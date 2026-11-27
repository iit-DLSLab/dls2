
#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <list>
#include <map>
#include <thread>
#include <queue>

#include <yaml-cpp/yaml.h>

#include "dls2/signal/writer.hpp"
#include "dls2/signal/reader.hpp"

namespace dls
{
	// Type-erased binding: "copy reader's msg into some object"
	class ReaderBindingBase {
	public:
		virtual ~ReaderBindingBase() = default;
		virtual void copyToField(void* target) = 0;
		virtual bool isValid() const = 0;
	};

	template <typename MsgT, typename TargetT>
	class ReaderBinding : public ReaderBindingBase {
	public:
		using ReaderPtrT = ReaderPtr<MsgT>;

		ReaderBinding(const ReaderPtrT& reader, MsgT TargetT::* field)
			: reader_(reader), field_(field) {}

		void copyToField(void* target) override {
			auto* typed = static_cast<TargetT*>(target);
			typed->*field_ = reader_->msg;
		}

		bool isValid() const override {
			return static_cast<bool>(reader_);
		}

	private:
		ReaderPtrT reader_;
		MsgT TargetT::* field_;
	};

	// Type-erased binding: "copy from some object into writer's msg"
	class WriterBindingBase {
	public:
		virtual ~WriterBindingBase() = default;
		virtual void copyFromField(const void* source) = 0;
		virtual bool isValid() const = 0;
	};

	template <typename MsgT, typename SourceT>
	class WriterBinding : public WriterBindingBase {
	public:
		using WriterPtrT = WriterPtr<MsgT>;

		WriterBinding(const WriterPtrT& writer, MsgT SourceT::* field)
			: writer_(writer), field_(field) {}

		void copyFromField(const void* source) override {
			auto* typed = static_cast<const SourceT*>(source);
			writer_->msg = typed->*field_;
		}

		bool isValid() const override {
			return static_cast<bool>(writer_);
		}

	private:
		WriterPtrT writer_;
		MsgT SourceT::* field_;
	};

	class TelemetryBase {

	public:
		
		explicit TelemetryBase(std::vector<std::shared_ptr<dls::ReaderBase>>& readers,
                  			   std::vector<std::shared_ptr<dls::WriterBase>>& writers);

		template <typename MsgT, typename TargetT>
		void bindReader(const ReaderPtr<MsgT>& reader, MsgT TargetT::* field);

		/**
		 * @brief Create a reader on topic and bind it like bindReader(reader, field). The ROS 2 type
		 * hash of the topic type is advertised by DDSParticipant::addReader.
		 */
		template <typename MsgT, typename TargetT>
		ReaderPtr<MsgT> bindReader(const std::shared_ptr<dls::DDSParticipant>& participant,
		                           const dls::topicType& topic,
		                           MsgT TargetT::* field,
		                           eprosima::fastdds::dds::DataReaderQos qos = eprosima::fastdds::dds::DATAREADER_QOS_DEFAULT);

		template <typename MsgT, typename SourceT>
		void bindWriter(const WriterPtr<MsgT>& writer, MsgT SourceT::* field);

		/**
		 * @brief Create a writer on topic and bind it like bindWriter(writer, field). The ROS 2 type
		 * hash of the topic type is advertised by DDSParticipant::addWriter.
		 */
		template <typename MsgT, typename SourceT>
		WriterPtr<MsgT> bindWriter(const std::shared_ptr<dls::DDSParticipant>& participant,
		                           const dls::topicType& topic,
		                           MsgT SourceT::* field,
		                           eprosima::fastdds::dds::DataWriterQos qos = eprosima::fastdds::dds::DATAWRITER_QOS_DEFAULT);

		template <typename InputT, typename OutputT>
    	void tick(InputT& input, OutputT& output);

	private:

		// References to OrchestratorBase-owned containers
		std::vector<std::shared_ptr<dls::ReaderBase>>& readers_;
		std::vector<std::shared_ptr<dls::WriterBase>>& writers_;

		std::vector<std::unique_ptr<ReaderBindingBase>> reader_bindings_;
		std::vector<std::unique_ptr<WriterBindingBase>> writer_bindings_;

	};
	
} // end namespace dls

#include "dls2/supervisor/telemetry_base.tpp"
